/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package com.android.imsstack.its.util.bodyhelper;

/**
 * A class containing XML templates with placeholders for Supplementary Service Control (SSC) tests.
 */
public class SscXmlTemplate {

    public static final boolean ENABLED = true;
    public static final boolean DISABLED = false;

    public static final String PRESENTATION_RESTRICTED = "presentation-restricted";
    public static final String PRESENTATION_NOT_RESTRICTED = "presentation-not-restricted";

    public static final String RULE_ID_BAOC_AUDIO = "call-barring-all-outgoing-audio";

    public static final String XMLNS_SS =
            " xmlns:ss=\"http://uri.etsi.org/ngn/params/xml/simservs/xcap\"";
    public static final String XMLNS_CP =
            " xmlns:cp=\"urn:ietf:params:xml:ns:common-policy\"";

    public static final String XMLNS_DECLS =
            " xmlns:SOAP-ENV=\"http://schemas.xmlsoap.org/soap/envelope/\""
            + " xmlns:SOAP-ENC=\"http://schemas.xmlsoap.org/soap/encoding/\""
            + " xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\""
            + " xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\""
            + " xmlns:cp=\"urn:ietf:params:xml:ns:common-policy\""
            + " xmlns:ss=\"http://uri.etsi.org/ngn/params/xml/simservs/xcap\""
            + " xmlns:ocp=\"urn:oma:xml:xdm:common-policy\""
            + " xmlns:utns=\"urn:com:att:tlv:utx\""
            + " xmlns:xe=\"urn:ietf:params:xml:ns:xcap-error\""
            + " xmlns:data=\"http://com/alu/icm/fs5000dbv5_0/data\""
            + " xmlns:prs=\"http://www.nokia.com/prs/SubscriptionAPI\"";

    public static final String ENTIRE_DOC_TEMPLATE =
            "<ss:simservs" + XMLNS_DECLS + ">"
            + "{cw_section}"
            + "{cf_section}"
            + "{cf_serv_cap}"
            + "{oip_section}"
            + "{oir_section}"
            + "{tip_section}"
            + "{tir_section}"
            + "{icb_section}"
            + "{ocb_section}"
            + "</ss:simservs>";

    // CW
    public static final String CW_TEMPLATE =
            "<ss:communication-waiting active=\"{cw_active}\"{xmlns_decls}>"
            + "</ss:communication-waiting>";

    // CF
    public static final String CF_SECTION_TEMPLATE =
            "<ss:communication-diversion active=\"{cf_active}\">"
            + "<ss:NoReplyTimer>{no_reply_timer}</ss:NoReplyTimer>"
            + "<cp:ruleset>"
            + "{cf_rules}"
            + "</cp:ruleset>"
            + "</ss:communication-diversion>";

    public static final String CF_RULE_TEMPLATE =
            "<cp:rule id=\"{rule_id}\">"
            + "<cp:conditions>"
            + "{rule_deactivated}"
            + "{condition}"
            + "{media}"
            + "</cp:conditions>"
            + "<cp:actions>"
            + "<ss:forward-to>"
            + "{target}"
            + "{extra_actions}"
            + "</ss:forward-to>"
            + "</cp:actions>"
            + "</cp:rule>";

    public static final String DEFAULT_CFU_EXTRA_ACTIONS =
            "<ss:notify-caller>true</ss:notify-caller>"
            + "<ss:reveal-identity-to-caller>true</ss:reveal-identity-to-caller>"
            + "<ss:reveal-served-user-identity-to-caller>false"
            + "</ss:reveal-served-user-identity-to-caller>"
            + "<ss:notify-served-user>false</ss:notify-served-user>"
            + "<ss:notify-served-user-on-outbound-call>false"
            + "</ss:notify-served-user-on-outbound-call>"
            + "<ss:reveal-identity-to-target>false</ss:reveal-identity-to-target>";

    public static final String DEFAULT_CF_EXTRA_ACTIONS =
            "<ss:notify-caller>true</ss:notify-caller>"
            + "<ss:reveal-identity-to-caller>true</ss:reveal-identity-to-caller>"
            + "<ss:reveal-served-user-identity-to-caller>false"
            + "</ss:reveal-served-user-identity-to-caller>"
            + "<ss:reveal-identity-to-target>false</ss:reveal-identity-to-target>";

    public static final String CF_QUERY_RESP_TEMPLATE =
            "<ss:communication-diversion active=\"true\""
            + XMLNS_CP + XMLNS_SS + ">"
            + "{no_reply_timer_tag}"
            + "<cp:ruleset>"
            + "{cf_rule}"
            + "</cp:ruleset>"
            + "</ss:communication-diversion>";

    public static final String CF_SERV_CAP_TEMPLATE =
            "<ss:communication-diversion-serv-cap active=\"true\">"
            + "<ss:serv-cap-conditions>"
            + "<ss:serv-cap-anonymous provisioned=\"false\"/>"
            + "<ss:serv-cap-busy provisioned=\"true\"/>"
            + "<ss:serv-cap-external-list provisioned=\"false\"/>"
            + "<ss:serv-cap-identity provisioned=\"false\"/>"
            + "<ss:serv-cap-media>"
            + "<ss:media>audio</ss:media>"
            + "<ss:media>video</ss:media>"
            + "</ss:serv-cap-media>"
            + "<ss:serv-cap-not-registered provisioned=\"false\"/>"
            + "<ss:serv-cap-no-answer provisioned=\"false\"/>"
            + "<ss:serv-cap-not-reachable provisioned=\"true\"/>"
            + "<ss:serv-cap-presence-status provisioned=\"false\"/>"
            + "<ss:serv-cap-rule-deactivated provisioned=\"true\"/>"
            + "<ss:serv-cap-selective provisioned=\"false\"/>"
            + "<ss:serv-cap-validity provisioned=\"false\"/>"
            + "<ss:serv-cap-default provisioned=\"true\"/>"
            + "</ss:serv-cap-conditions>"
            + "<ss:serv-cap-actions>"
            + "<ss:serv-cap-target>"
            + "<ss:telephony-type/>"
            + "</ss:serv-cap-target>"
            + "<ss:serv-cap-notify-caller provisioned=\"false\"/>"
            + "<ss:serv-cap-notify-served-user provisioned=\"false\"/>"
            + "<ss:serv-cap-notify-served-user-on-outbound-call provisioned=\"false\"/>"
            + "<ss:serv-cap-reveal-identity-to-caller provisioned=\"false\"/>"
            + "<ss:serv-cap-reveal-served-user-identity-to-caller provisioned=\"false\"/>"
            + "<ss:serv-cap-reveal-identity-to-target provisioned=\"false\"/>"
            + "</ss:serv-cap-actions>"
            + "</ss:communication-diversion-serv-cap>";

    // LID (OIP, OIR, TIP, TIR)
    public static final String OIP_TEMPLATE =
            "<ss:originating-identity-presentation active=\"{oip_active}\"{xmlns_decls}/>";

    public static final String OIR_TEMPLATE =
            "<ss:originating-identity-presentation-restriction "
            + "active=\"{oir_active}\"{xmlns_decls}>"
            + "<ss:default-behaviour>{oir_default_behaviour}</ss:default-behaviour>"
            + "</ss:originating-identity-presentation-restriction>";

    public static final String TIP_TEMPLATE =
            "<ss:terminating-identity-presentation active=\"{tip_active}\"{xmlns_decls}/>";

    public static final String TIR_TEMPLATE =
            "<ss:terminating-identity-presentation-restriction "
            + "active=\"{tir_active}\"{xmlns_decls}>"
            + "<ss:default-behaviour>{tir_default_behaviour}</ss:default-behaviour>"
            + "</ss:terminating-identity-presentation-restriction>";

    // ICB
    public static final String ICB_SECTION_TEMPLATE =
            "<ss:incoming-communication-barring active=\"{icb_active}\">"
            + "<cp:ruleset>"
            + "{icb_rules}"
            + "</cp:ruleset>"
            + "</ss:incoming-communication-barring>";

    public static final String ICB_RULE_TEMPLATE =
            "<cp:rule id=\"{rule_id}\">"
            + "<cp:conditions>"
            + "{rule_deactivated}"
            + "{condition}"
            + "{media}"
            + "</cp:conditions>"
            + "<cp:actions>"
            + "<ss:allow>false</ss:allow>"
            + "</cp:actions>"
            + "</cp:rule>";

    public static final String ICB_QUERY_RESP_TEMPLATE =
            "<ss:incoming-communication-barring active=\"true\""
            + XMLNS_CP + XMLNS_SS + ">"
            + "<cp:ruleset>"
            + "{icb_rule}"
            + "</cp:ruleset>"
            + "</ss:incoming-communication-barring>";

    // OCB
    public static final String OCB_SECTION_TEMPLATE =
            "<ss:outgoing-communication-barring active=\"{ocb_active}\">"
            + "<cp:ruleset>"
            + "{ocb_rules}"
            + "</cp:ruleset>"
            + "</ss:outgoing-communication-barring>";

    public static final String OCB_RULE_TEMPLATE =
            "<cp:rule id=\"{rule_id}\">"
            + "<cp:conditions>"
            + "{rule_deactivated}"
            + "{condition}"
            + "{media}"
            + "</cp:conditions>"
            + "<cp:actions>"
            + "<ss:allow>false</ss:allow>"
            + "</cp:actions>"
            + "</cp:rule>";

    public static final String OCB_QUERY_RESP_TEMPLATE =
            "<ss:outgoing-communication-barring active=\"true\""
            + XMLNS_CP + XMLNS_SS + ">"
            + "<cp:ruleset>"
            + "{ocb_rule}"
            + "</cp:ruleset>"
            + "</ss:outgoing-communication-barring>";
}
